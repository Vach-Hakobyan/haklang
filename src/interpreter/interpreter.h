#ifndef HAKLANG_INTERPRETER_H
#define HAKLANG_INTERPRETER_H
#include "../ast/ast.h"
#include "../runtime/environment.h"
#ifndef HAKLANG_MAX_CALL_DEPTH
#define HAKLANG_MAX_CALL_DEPTH 128
#endif
#if HAKLANG_MAX_CALL_DEPTH < 1
#error "HAKLANG_MAX_CALL_DEPTH must be at least 1"
#endif
typedef struct {
    Environment env;
    const char *file;
    int failed;
    int control;
    int loop_depth;
    size_t call_depth;
    int function_depth;
    int returning;
    Value return_value;
#ifdef HAKLANG_TEST_ALLOC
    int suppress_diagnostics;
#endif
} Interpreter;
void interpreter_init(Interpreter*i,const char*file); int interpreter_run(Interpreter*i,Stmt*s); void interpreter_free(Interpreter*i);
#endif
