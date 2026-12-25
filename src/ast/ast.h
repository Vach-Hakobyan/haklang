#ifndef HAKLANG_AST_H
#define HAKLANG_AST_H
#include "../lexer/lexer.h"
typedef enum { AST_NUMBER, AST_STRING, AST_BOOL, AST_NULL, AST_VARIABLE, AST_UNARY, AST_BINARY, AST_CALL, AST_ARRAY, AST_INDEX, AST_PROPERTY, AST_METHOD, AST_OBJECT } ExprKind;
typedef struct Expr Expr;
struct Expr { ExprKind kind; Token token; double number; char *text; int boolean; TokenType op; Expr *left,*right; Expr **args; size_t arg_count; char **keys; };
typedef enum { ST_BLOCK, ST_DECL, ST_SHOW, ST_ASSIGN, ST_CHECK, ST_WHILE, ST_LOOP, ST_BREAK, ST_CONTINUE, ST_EXPR, ST_FUNCTION, ST_GIVE, ST_INDEX_ASSIGN, ST_PROPERTY_ASSIGN } StmtKind;
typedef struct Stmt Stmt;
struct Stmt { StmtKind kind; Token token; char *name; int fixed; TokenType op; Expr *expr; Expr *target; Stmt *step; Stmt **items; size_t count; char **params; size_t param_count; Stmt *body,*alternative,*init; };
void expr_free(Expr *e); void stmt_free(Stmt *s);
#endif
