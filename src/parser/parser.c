#include "parser.h"

#include "../utils/alloc.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void parser_error(Parser *parser, Token token, const char *message) {
    if (!parser->failed
#ifdef HAKLANG_TEST_ALLOC
        && !parser->suppress_diagnostics
#endif
    )
        fprintf(stderr, "%s:%d:%d: %s\n", parser->file, token.line,
                token.column, message);
    parser->failed = 1;
}

static void parser_oom(Parser *parser, Token token) {
    parser_error(parser, token, "out of memory while parsing");
}

static void advance(Parser *parser) {
    if (parser->failed) return;
    parser->current = lexer_next(&parser->lexer);
    if (parser->current.type == TOKEN_ERROR)
        parser_error(parser, parser->current, "invalid token");
}

static int accept(Parser *parser, TokenType type) {
    if (parser->failed || parser->current.type != type) return 0;
    advance(parser);
    return 1;
}

static int next_char_is(Parser *parser, char c) {
    size_t index = parser->lexer.current;
    while (index < parser->lexer.length &&
           isspace((unsigned char)parser->lexer.source[index])) index++;
    return index < parser->lexer.length && parser->lexer.source[index] == c;
}

static int expect(Parser *parser, TokenType type) {
    if (accept(parser, type)) return 1;
    if (!parser->failed) {
        char message[96];
        snprintf(message, sizeof message, "expected %s", token_type_name(type));
        parser_error(parser, parser->current, message);
    }
    return 0;
}

static char *copy_bytes(Parser *parser, Token token, const char *text,
                        size_t length) {
    if (length == SIZE_MAX) {
        parser_oom(parser, token);
        return NULL;
    }
    char *copy = hk_malloc(length + 1);
    if (!copy) {
        parser_oom(parser, token);
        return NULL;
    }
    if (length) memcpy(copy, text, length);
    copy[length] = '\0';
    return copy;
}

static Expr *node(Parser *parser, ExprKind kind, Token token) {
    Expr *expression = hk_calloc(1, sizeof *expression);
    if (!expression) {
        parser_oom(parser, token);
        return NULL;
    }
    expression->kind = kind;
    expression->token = token;
    return expression;
}

static Stmt *statement_node(Parser *parser, StmtKind kind, Token token) {
    Stmt *statement = hk_calloc(1, sizeof *statement);
    if (!statement) {
        parser_oom(parser, token);
        return NULL;
    }
    statement->kind = kind;
    statement->token = token;
    return statement;
}

static int append_expr(Parser *parser, Expr *expression, Expr *item,
                       Token token) {
    if (expression->arg_count >= SIZE_MAX / sizeof *expression->args) {
        parser_oom(parser, token);
        return 0;
    }
    size_t count = expression->arg_count + 1;
    Expr **items = hk_realloc(expression->args, count * sizeof *items);
    if (!items) {
        parser_oom(parser, token);
        return 0;
    }
    expression->args = items;
    expression->args[expression->arg_count++] = item;
    return 1;
}

static int append_object_entry(Parser *parser, Expr *expression, char *key,
                               Expr *value, Token token) {
    if (expression->arg_count >= SIZE_MAX / sizeof *expression->args ||
        expression->arg_count >= SIZE_MAX / sizeof *expression->keys) {
        parser_oom(parser, token);
        return 0;
    }
    size_t count = expression->arg_count + 1;
    Expr **values = hk_realloc(expression->args, count * sizeof *values);
    if (!values) {
        parser_oom(parser, token);
        return 0;
    }
    expression->args = values;
    char **keys = hk_realloc(expression->keys, count * sizeof *keys);
    if (!keys) {
        parser_oom(parser, token);
        return 0;
    }
    expression->keys = keys;
    expression->args[expression->arg_count] = value;
    expression->keys[expression->arg_count] = key;
    expression->arg_count = count;
    return 1;
}

static int append_stmt(Parser *parser, Stmt *block, Stmt *item, Token token) {
    if (block->count >= SIZE_MAX / sizeof *block->items) {
        parser_oom(parser, token);
        return 0;
    }
    size_t count = block->count + 1;
    Stmt **items = hk_realloc(block->items, count * sizeof *items);
    if (!items) {
        parser_oom(parser, token);
        return 0;
    }
    block->items = items;
    block->items[block->count++] = item;
    return 1;
}

static int append_parameter(Parser *parser, Stmt *function, char *name,
                            Token token) {
    for (size_t i = 0; i < function->param_count; ++i) {
        if (strcmp(function->params[i], name) == 0) {
            char message[160];
            snprintf(message, sizeof message, "duplicate parameter '%s'", name);
            parser_error(parser, token, message);
            free(name);
            return 0;
        }
    }
    if (function->param_count >= SIZE_MAX / sizeof *function->params) {
        parser_oom(parser, token);
        free(name);
        return 0;
    }
    size_t count = function->param_count + 1;
    char **params = hk_realloc(function->params, count * sizeof *params);
    if (!params) {
        parser_oom(parser, token);
        free(name);
        return 0;
    }
    function->params = params;
    function->params[function->param_count++] = name;
    return 1;
}

static Expr *parse_expr(Parser *parser);
static Stmt *parse_statement(Parser *parser);

static Expr *parse_argument_list(Parser *parser, Expr *call, Token token) {
    if (parser->current.type != TOKEN_RIGHT_PAREN) {
        do {
            Expr *argument = parse_expr(parser);
            if (!argument || !append_expr(parser, call, argument, token)) {
                expr_free(argument);
                expr_free(call);
                return NULL;
            }
        } while (accept(parser, TOKEN_COMMA));
    }
    expect(parser, TOKEN_RIGHT_PAREN);
    return call;
}

static Expr *parse_object(Parser *parser, Token token) {
    Expr *object = node(parser, AST_OBJECT, token);
    if (!object) return NULL;
    advance(parser);
    if (parser->current.type != TOKEN_RIGHT_BRACE) {
        do {
            Token key_token = parser->current;
            if (key_token.type != TOKEN_IDENTIFIER && key_token.type != TOKEN_STRING) {
                parser_error(parser, key_token, "expected object property name");
                break;
            }
            size_t key_length = key_token.type == TOKEN_STRING
                                    ? key_token.length - 2 : key_token.length;
            const char *key_text = key_token.lexeme +
                                   (key_token.type == TOKEN_STRING ? 1 : 0);
            char *key = copy_bytes(parser, key_token, key_text, key_length);
            if (!key) break;
            for (size_t i = 0; i < object->arg_count; ++i) {
                if (strcmp(object->keys[i], key) == 0) {
                    char message[200];
                    snprintf(message, sizeof message, "duplicate object key '%s'", key);
                    parser_error(parser, key_token, message);
                    break;
                }
            }
            if (parser->failed) {
                free(key);
                break;
            }
            advance(parser);
            if (!expect(parser, TOKEN_COLON)) {
                free(key);
                break;
            }
            Expr *value = parse_expr(parser);
            if (!value || !append_object_entry(parser, object, key, value, key_token)) {
                free(key);
                expr_free(value);
                break;
            }
        } while (accept(parser, TOKEN_COMMA));
    }
    expect(parser, TOKEN_RIGHT_BRACE);
    if (parser->failed) {
        expr_free(object);
        return NULL;
    }
    return object;
}

static Expr *primary(Parser *parser) {
    Token token = parser->current;
    Expr *expression;
    if (parser->failed) return NULL;
    if (accept(parser, TOKEN_LEFT_PAREN)) {
        expression = parse_expr(parser);
        expect(parser, TOKEN_RIGHT_PAREN);
        return expression;
    }
    if (token.type == TOKEN_NUMBER) {
        expression = node(parser, AST_NUMBER, token);
        if (!expression) return NULL;
        char *number_text = copy_bytes(parser, token, token.lexeme, token.length);
        if (!number_text) {
            expr_free(expression);
            return NULL;
        }
        expression->number = strtod(number_text, NULL);
        free(number_text);
        advance(parser);
        return expression;
    }
    if (token.type == TOKEN_STRING) {
        expression = node(parser, AST_STRING, token);
        if (!expression) return NULL;
        if (token.length < 2) {
            parser_error(parser, token, "invalid string literal");
            expr_free(expression);
            return NULL;
        }
        expression->text = copy_bytes(parser, token, token.lexeme + 1,
                                      token.length - 2);
        if (!expression->text) {
            expr_free(expression);
            return NULL;
        }
        advance(parser);
        return expression;
    }
    if (token.type == TOKEN_TRUE || token.type == TOKEN_FALSE) {
        expression = node(parser, AST_BOOL, token);
        if (!expression) return NULL;
        expression->boolean = token.type == TOKEN_TRUE;
        advance(parser);
        return expression;
    }
    if (token.type == TOKEN_NULL) {
        expression = node(parser, AST_NULL, token);
        if (!expression) return NULL;
        advance(parser);
        return expression;
    }
    if (token.type == TOKEN_LEFT_BRACE) return parse_object(parser, token);
    if (token.type == TOKEN_LEFT_BRACKET) {
        expression = node(parser, AST_ARRAY, token);
        if (!expression) return NULL;
        advance(parser);
        if (parser->current.type != TOKEN_RIGHT_BRACKET) {
            do {
                Expr *item = parse_expr(parser);
                if (!item || !append_expr(parser, expression, item, token)) {
                    expr_free(item);
                    expr_free(expression);
                    return NULL;
                }
            } while (accept(parser, TOKEN_COMMA));
        }
        expect(parser, TOKEN_RIGHT_BRACKET);
        if (parser->failed) {
            expr_free(expression);
            return NULL;
        }
        return expression;
    }
    if (token.type == TOKEN_ASK || token.type == TOKEN_IDENTIFIER) {
        advance(parser);
        if (accept(parser, TOKEN_LEFT_PAREN)) {
            expression = node(parser, AST_CALL, token);
            if (!expression) return NULL;
            if (token.type == TOKEN_ASK)
                expression->text = copy_bytes(parser, token, "ask", 3);
            else
                expression->text = copy_bytes(parser, token, token.lexeme,
                                              token.length);
            if (!expression->text) {
                expr_free(expression);
                return NULL;
            }
            return parse_argument_list(parser, expression, token);
        }
        if (token.type == TOKEN_ASK) {
            parser_error(parser, token, "expected ( after ask");
            return NULL;
        }
        expression = node(parser, AST_VARIABLE, token);
        if (!expression) return NULL;
        expression->text = copy_bytes(parser, token, token.lexeme, token.length);
        if (!expression->text) {
            expr_free(expression);
            return NULL;
        }
        return expression;
    }
    if (token.type == TOKEN_BANG || token.type == TOKEN_MINUS) {
        advance(parser);
        expression = node(parser, AST_UNARY, token);
        if (!expression) return NULL;
        expression->op = token.type;
        expression->left = primary(parser);
        if (parser->failed || !expression->left) {
            expr_free(expression);
            return NULL;
        }
        return expression;
    }
    parser_error(parser, token, "expected expression");
    return NULL;
}

static Expr *postfix(Parser *parser) {
    Expr *expression = primary(parser);
    if (!expression) return NULL;
    for (;;) {
        if (accept(parser, TOKEN_LEFT_BRACKET)) {
            Token token = expression->token;
            Expr *index = node(parser, AST_INDEX, token);
            if (!index) {
                expr_free(expression);
                return NULL;
            }
            index->left = expression;
            index->right = parse_expr(parser);
            expect(parser, TOKEN_RIGHT_BRACKET);
            if (parser->failed || !index->right) {
                expr_free(index);
                return NULL;
            }
            expression = index;
            continue;
        }
        if (accept(parser, TOKEN_DOT)) {
            Token name = parser->current;
            if (name.type != TOKEN_IDENTIFIER) {
                expect(parser, TOKEN_IDENTIFIER);
                expr_free(expression);
                return NULL;
            }
            advance(parser);
            Expr *property;
            if (accept(parser, TOKEN_LEFT_PAREN)) {
                property = node(parser, AST_METHOD, name);
                if (!property) {
                    expr_free(expression);
                    return NULL;
                }
                property->left = expression;
                property->text = copy_bytes(parser, name, name.lexeme, name.length);
                if (!property->text) {
                    expr_free(property);
                    return NULL;
                }
                if (parser->current.type != TOKEN_RIGHT_PAREN) {
                    do {
                        Expr *argument = parse_expr(parser);
                        if (!argument || !append_expr(parser, property, argument, name)) {
                            expr_free(argument);
                            expr_free(property);
                            return NULL;
                        }
                    } while (accept(parser, TOKEN_COMMA));
                }
                expect(parser, TOKEN_RIGHT_PAREN);
                if (parser->failed) {
                    expr_free(property);
                    return NULL;
                }
            } else {
                property = node(parser, AST_PROPERTY, name);
                if (!property) {
                    expr_free(expression);
                    return NULL;
                }
                property->left = expression;
                property->text = copy_bytes(parser, name, name.lexeme, name.length);
                if (!property->text) {
                    expr_free(property);
                    return NULL;
                }
            }
            expression = property;
            continue;
        }
        return expression;
    }
}

static Expr *binary(Parser *parser, Expr *(*subparser)(Parser *),
                    const TokenType *operators, size_t operator_count) {
    Expr *left = subparser(parser);
    if (!left || parser->failed) return left;
    for (;;) {
        size_t index;
        for (index = 0; index < operator_count &&
             parser->current.type != operators[index]; ++index) {}
        if (index == operator_count || parser->failed) return left;
        Token token = parser->current;
        advance(parser);
        Expr *right = subparser(parser);
        if (!right || parser->failed) {
            expr_free(left);
            expr_free(right);
            return NULL;
        }
        Expr *combined = node(parser, AST_BINARY, token);
        if (!combined) {
            expr_free(left);
            expr_free(right);
            return NULL;
        }
        combined->op = token.type;
        combined->left = left;
        combined->right = right;
        left = combined;
    }
}

static Expr *multiplication(Parser *parser) {
    static const TokenType operators[] = {TOKEN_STAR, TOKEN_SLASH, TOKEN_PERCENT};
    return binary(parser, postfix, operators, sizeof operators / sizeof operators[0]);
}

static Expr *addition(Parser *parser) {
    static const TokenType operators[] = {TOKEN_PLUS, TOKEN_MINUS};
    return binary(parser, multiplication, operators, sizeof operators / sizeof operators[0]);
}

static Expr *comparison(Parser *parser) {
    static const TokenType operators[] = {
        TOKEN_EQUAL_EQUAL, TOKEN_BANG_EQUAL, TOKEN_GREATER, TOKEN_LESS,
        TOKEN_GREATER_EQUAL, TOKEN_LESS_EQUAL
    };
    return binary(parser, addition, operators, sizeof operators / sizeof operators[0]);
}

static Expr *logical_and(Parser *parser) {
    static const TokenType operators[] = {TOKEN_AND_AND};
    return binary(parser, comparison, operators, sizeof operators / sizeof operators[0]);
}

static Expr *parse_expr(Parser *parser) {
    static const TokenType operators[] = {TOKEN_OR_OR};
    return binary(parser, logical_and, operators, sizeof operators / sizeof operators[0]);
}

static Stmt *block(Parser *parser, Token token) {
    Stmt *result = statement_node(parser, ST_BLOCK, token);
    if (!result) return NULL;
    if (!expect(parser, TOKEN_LEFT_BRACE)) {
        stmt_free(result);
        return NULL;
    }
    while (!parser->failed && parser->current.type != TOKEN_RIGHT_BRACE &&
           parser->current.type != TOKEN_EOF) {
        Stmt *item = parse_statement(parser);
        if (!item || !append_stmt(parser, result, item, token)) {
            stmt_free(item);
            stmt_free(result);
            return NULL;
        }
    }
    expect(parser, TOKEN_RIGHT_BRACE);
    if (parser->failed) {
        stmt_free(result);
        return NULL;
    }
    return result;
}

static Stmt *parse_declaration(Parser *parser, Token token, int fixed) {
    Stmt *result = statement_node(parser, ST_DECL, token);
    if (!result) return NULL;
    result->fixed = fixed;
    if (parser->current.type != TOKEN_IDENTIFIER) {
        expect(parser, TOKEN_IDENTIFIER);
        stmt_free(result);
        return NULL;
    }
    Token name = parser->current;
    result->name = copy_bytes(parser, name, name.lexeme, name.length);
    if (!result->name) {
        stmt_free(result);
        return NULL;
    }
    advance(parser);
    expect(parser, TOKEN_EQUAL);
    result->expr = parse_expr(parser);
    if (parser->failed || !result->expr) {
        stmt_free(result);
        return NULL;
    }
    return result;
}

static Stmt *parse_function(Parser *parser, Token token) {
    Stmt *function = statement_node(parser, ST_FUNCTION, token);
    if (!function) return NULL;
    if (parser->current.type != TOKEN_IDENTIFIER) {
        expect(parser, TOKEN_IDENTIFIER);
        stmt_free(function);
        return NULL;
    }
    Token name = parser->current;
    function->name = copy_bytes(parser, name, name.lexeme, name.length);
    if (!function->name) {
        stmt_free(function);
        return NULL;
    }
    advance(parser);
    if (!expect(parser, TOKEN_LEFT_PAREN)) {
        stmt_free(function);
        return NULL;
    }
    if (parser->current.type != TOKEN_RIGHT_PAREN) {
        do {
            Token parameter = parser->current;
            if (parameter.type != TOKEN_IDENTIFIER) {
                expect(parser, TOKEN_IDENTIFIER);
                stmt_free(function);
                return NULL;
            }
            char *parameter_name = copy_bytes(parser, parameter,
                                              parameter.lexeme, parameter.length);
            if (!parameter_name || !append_parameter(parser, function,
                                                      parameter_name, parameter)) {
                if (parameter_name && !parser->failed) free(parameter_name);
                stmt_free(function);
                return NULL;
            }
            advance(parser);
        } while (accept(parser, TOKEN_COMMA));
    }
    if (!expect(parser, TOKEN_RIGHT_PAREN)) {
        stmt_free(function);
        return NULL;
    }
    function->body = block(parser, token);
    if (!function->body) {
        stmt_free(function);
        return NULL;
    }
    return function;
}

static Stmt *parse_loop(Parser *parser, Token token) {
    Stmt *loop = statement_node(parser, ST_LOOP, token);
    if (!loop) return NULL;
    if (!expect(parser, TOKEN_LEFT_PAREN)) goto failed;
    Token name = parser->current;
    if (name.type == TOKEN_MAKE || name.type == TOKEN_FIXED) {
        advance(parser);
        name = parser->current;
    }
    if (name.type != TOKEN_IDENTIFIER) {
        expect(parser, TOKEN_IDENTIFIER);
        goto failed;
    }
    loop->init = statement_node(parser, ST_DECL, name);
    if (!loop->init) goto failed;
    loop->init->name = copy_bytes(parser, name, name.lexeme, name.length);
    if (!loop->init->name) goto failed;
    advance(parser);
    if (!expect(parser, TOKEN_EQUAL)) goto failed;
    loop->init->expr = parse_expr(parser);
    if (!loop->init->expr || !expect(parser, TOKEN_SEMICOLON)) goto failed;
    loop->expr = parse_expr(parser);
    if (!loop->expr || !expect(parser, TOKEN_SEMICOLON)) goto failed;
    if (parser->current.type == TOKEN_IDENTIFIER) {
        Token step_name = parser->current;
        loop->step = statement_node(parser, ST_ASSIGN, step_name);
        if (!loop->step) goto failed;
        loop->step->name = copy_bytes(parser, step_name, step_name.lexeme,
                                      step_name.length);
        if (!loop->step->name) goto failed;
        advance(parser);
        loop->step->op = parser->current.type;
        if (loop->step->op == TOKEN_PLUS_PLUS || loop->step->op == TOKEN_MINUS_MINUS) {
            loop->step->op = loop->step->op == TOKEN_PLUS_PLUS
                                 ? TOKEN_PLUS_EQUAL : TOKEN_MINUS_EQUAL;
            advance(parser);
            loop->step->expr = node(parser, AST_NUMBER, step_name);
            if (!loop->step->expr) goto failed;
            loop->step->expr->number = 1;
        } else {
            advance(parser);
            loop->step->expr = parse_expr(parser);
            if (!loop->step->expr) goto failed;
        }
    }
    if (!expect(parser, TOKEN_RIGHT_PAREN)) goto failed;
    loop->body = block(parser, token);
    if (!loop->body) goto failed;
    return loop;

failed:
    stmt_free(loop);
    return NULL;
}

static Stmt *parse_identifier_statement(Parser *parser, Token token) {
    advance(parser);
    if (parser->current.type == TOKEN_LEFT_PAREN) {
        parser->current = token;
        parser->lexer.current = (size_t)(token.lexeme - parser->lexer.source);
        parser->lexer.line = token.line;
        parser->lexer.column = token.column;
        advance(parser);
        Stmt *result = statement_node(parser, ST_EXPR, token);
        if (!result) return NULL;
        result->expr = parse_expr(parser);
        if (!result->expr) {
            stmt_free(result);
            return NULL;
        }
        return result;
    }
    if (parser->current.type == TOKEN_DOT) {
        parser->current = token;
        parser->lexer.current = (size_t)(token.lexeme - parser->lexer.source);
        parser->lexer.line = token.line;
        parser->lexer.column = token.column;
        advance(parser);
        Expr *target = parse_expr(parser);
        if (!target) return NULL;
        if (accept(parser, TOKEN_EQUAL)) {
            Stmt *result = statement_node(parser, ST_PROPERTY_ASSIGN, token);
            if (!result) {
                expr_free(target);
                return NULL;
            }
            result->target = target;
            result->expr = parse_expr(parser);
            if (!result->expr) {
                stmt_free(result);
                return NULL;
            }
            return result;
        }
        Stmt *result = statement_node(parser, ST_EXPR, token);
        if (!result) {
            expr_free(target);
            return NULL;
        }
        result->expr = target;
        return result;
    }

    Stmt *result = statement_node(parser, ST_ASSIGN, token);
    if (!result) return NULL;
    result->name = copy_bytes(parser, token, token.lexeme, token.length);
    if (!result->name) {
        stmt_free(result);
        return NULL;
    }
    result->op = parser->current.type;
    if (result->op == TOKEN_PLUS_PLUS || result->op == TOKEN_MINUS_MINUS) {
        advance(parser);
        result->expr = node(parser, AST_NUMBER, token);
        if (!result->expr) {
            stmt_free(result);
            return NULL;
        }
        result->expr->number = 1;
        result->op = result->op == TOKEN_PLUS_PLUS ? TOKEN_PLUS_EQUAL
                                                   : TOKEN_MINUS_EQUAL;
        return result;
    }
    if (result->op != TOKEN_EQUAL && result->op != TOKEN_PLUS_EQUAL &&
        result->op != TOKEN_MINUS_EQUAL && result->op != TOKEN_STAR_EQUAL &&
        result->op != TOKEN_SLASH_EQUAL) {
        parser_error(parser, token, "invalid assignment");
        stmt_free(result);
        return NULL;
    }
    advance(parser);
    result->expr = parse_expr(parser);
    if (!result->expr) {
        stmt_free(result);
        return NULL;
    }
    return result;
}

static Stmt *parse_statement(Parser *parser) {
    Token token = parser->current;
    if (parser->failed) return NULL;
    if (accept(parser, TOKEN_MAKE)) return parse_declaration(parser, token, 0);
    if (accept(parser, TOKEN_FIXED)) return parse_declaration(parser, token, 1);
    if (accept(parser, TOKEN_SHOW)) {
        Stmt *result = statement_node(parser, ST_SHOW, token);
        if (!result) return NULL;
        result->expr = parse_expr(parser);
        while (result->expr && accept(parser, TOKEN_COMMA)) {
            Expr *right = parse_expr(parser);
            Expr *combined = node(parser, AST_BINARY, token);
            if (!right || !combined) {
                expr_free(right);
                expr_free(combined);
                stmt_free(result);
                return NULL;
            }
            combined->op = TOKEN_PLUS;
            combined->left = result->expr;
            combined->right = right;
            result->expr = combined;
        }
        if (!result->expr || parser->failed) {
            stmt_free(result);
            return NULL;
        }
        return result;
    }
    if (accept(parser, TOKEN_CHECK)) {
        Stmt *result = statement_node(parser, ST_CHECK, token);
        if (!result) return NULL;
        if (!expect(parser, TOKEN_LEFT_PAREN)) goto check_failed;
        result->expr = parse_expr(parser);
        if (!result->expr || !expect(parser, TOKEN_RIGHT_PAREN)) goto check_failed;
        result->body = block(parser, token);
        if (!result->body) goto check_failed;
        if (accept(parser, TOKEN_OTHERWISE)) {
            result->alternative = parser->current.type == TOKEN_CHECK
                                      ? parse_statement(parser) : block(parser, token);
            if (!result->alternative) goto check_failed;
        }
        return result;
check_failed:
        stmt_free(result);
        return NULL;
    }
    if (accept(parser, TOKEN_GIVE)) {
        Stmt *result = statement_node(parser, ST_GIVE, token);
        if (!result) return NULL;
        result->expr = parse_expr(parser);
        if (!result->expr) {
            stmt_free(result);
            return NULL;
        }
        return result;
    }
    if (accept(parser, TOKEN_CREATE)) return parse_function(parser, token);
    if (accept(parser, TOKEN_WHILE)) {
        Stmt *result = statement_node(parser, ST_WHILE, token);
        if (!result) return NULL;
        if (!expect(parser, TOKEN_LEFT_PAREN)) goto while_failed;
        result->expr = parse_expr(parser);
        if (!result->expr || !expect(parser, TOKEN_RIGHT_PAREN)) goto while_failed;
        result->body = block(parser, token);
        if (!result->body) goto while_failed;
        return result;
while_failed:
        stmt_free(result);
        return NULL;
    }
    if (accept(parser, TOKEN_LOOP)) return parse_loop(parser, token);
    if (accept(parser, TOKEN_BREAK)) return statement_node(parser, ST_BREAK, token);
    if (accept(parser, TOKEN_CONTINUE)) return statement_node(parser, ST_CONTINUE, token);
    if (parser->current.type == TOKEN_IDENTIFIER && next_char_is(parser, '[')) {
        advance(parser);
        Expr *base = node(parser, AST_VARIABLE, token);
        if (!base) return NULL;
        base->text = copy_bytes(parser, token, token.lexeme, token.length);
        if (!base->text) {
            expr_free(base);
            return NULL;
        }
        if (!expect(parser, TOKEN_LEFT_BRACKET)) {
            expr_free(base);
            return NULL;
        }
        Expr *target = node(parser, AST_INDEX, token);
        if (!target) {
            expr_free(base);
            return NULL;
        }
        target->left = base;
        target->right = parse_expr(parser);
        if (!target->right || !expect(parser, TOKEN_RIGHT_BRACKET)) {
            expr_free(target);
            return NULL;
        }
        Stmt *result = statement_node(parser, ST_INDEX_ASSIGN, token);
        if (!result) {
            expr_free(target);
            return NULL;
        }
        result->target = target;
        if (!expect(parser, TOKEN_EQUAL)) {
            stmt_free(result);
            return NULL;
        }
        result->expr = parse_expr(parser);
        if (!result->expr) {
            stmt_free(result);
            return NULL;
        }
        return result;
    }
    if (parser->current.type == TOKEN_IDENTIFIER)
        return parse_identifier_statement(parser, token);
    if (parser->current.type == TOKEN_LEFT_BRACE)
        return block(parser, token);
    parser_error(parser, token, "unsupported statement");
    return NULL;
}

void parser_init(Parser *parser, const char *source, size_t length,
                 const char *file) {
    memset(parser, 0, sizeof *parser);
    parser->file = file;
    lexer_init(&parser->lexer, source, length, file);
    advance(parser);
}

Stmt *parser_program(Parser *parser) {
    Token token = parser->current;
    Stmt *program = statement_node(parser, ST_BLOCK, token);
    if (!program) return NULL;
    while (!parser->failed && parser->current.type != TOKEN_EOF) {
        Token statement_token = parser->current;
        Stmt *item = parse_statement(parser);
        if (!item || !append_stmt(parser, program, item, statement_token)) {
            stmt_free(item);
            stmt_free(program);
            return NULL;
        }
    }
    if (parser->failed) {
        stmt_free(program);
        return NULL;
    }
    return program;
}
