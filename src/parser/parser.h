#ifndef HAKLANG_PARSER_H
#define HAKLANG_PARSER_H
#include "../ast/ast.h"
typedef struct {
    Lexer lexer;
    Token current;
    const char *file;
    int failed;
#ifdef HAKLANG_TEST_ALLOC
    int suppress_diagnostics;
#endif
} Parser;
void parser_init(Parser*p,const char*s,size_t n,const char*file);
Stmt *parser_program(Parser*p);
#endif
