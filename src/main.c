#include "utils/alloc.h"
#include "parser/parser.h"
#include "interpreter/interpreter.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static char *read_line(FILE *stream, size_t *length, int *out_of_memory) {
    size_t cap=128,n=0;char *line=hk_malloc(cap);if(!line){*out_of_memory=1;return NULL;}int ch;
    while((ch=fgetc(stream))!=EOF&&ch!='\n'){
        if(n+1>=cap){if(cap>(size_t)-1/2){free(line);*out_of_memory=1;return NULL;}size_t next=cap*2;char*p=hk_realloc(line,next);if(!p){free(line);*out_of_memory=1;return NULL;}line=p;cap=next;}
        line[n++]=(char)ch;
    }
    if(ch==EOF&&n==0){free(line);return NULL;}line[n]=0;*length=n;return line;
}
static int needs_more(const char *source) {
    size_t parentheses = 0, brackets = 0, braces = 0;
    int quote = 0, escape = 0;
    for (; *source; ++source) {
        char c = *source;
        if (quote) {
            if (escape) escape = 0;
            else if (c == '\\') escape = 1;
            else if (c == quote) quote = 0;
            continue;
        }
        if (c == '"' || c == '\'') { quote = c; continue; }
        if (c == '(') parentheses++;
        else if (c == ')' && parentheses) parentheses--;
        else if (c == '[') brackets++;
        else if (c == ']' && brackets) brackets--;
        else if (c == '{') braces++;
        else if (c == '}' && braces) braces--;
    }
    return quote || parentheses || brackets || braces;
}
static int execute(Interpreter*i,const char*source,size_t n,const char*file){Parser p;parser_init(&p,source,n,file);Stmt*tree=parser_program(&p);int ok=!p.failed&&interpreter_run(i,tree);stmt_free(tree);return ok;}
static int contains_function(Stmt *statement) {
    if (!statement) return 0;
    if (statement->kind == ST_FUNCTION) return 1;
    if (contains_function(statement->body) ||
        contains_function(statement->alternative) ||
        contains_function(statement->init) ||
        contains_function(statement->step)) return 1;
    for (size_t i = 0; i < statement->count; ++i)
        if (contains_function(statement->items[i])) return 1;
    return 0;
}

static int process_repl_command(Interpreter *interpreter, const char *source,
                                size_t length, Stmt ***trees,
                                size_t *tree_count, size_t *tree_capacity) {
    Parser parser;
    parser_init(&parser, source, length, "<repl>");
    Stmt *tree = parser_program(&parser);
    if (parser.failed) {
        stmt_free(tree);
        return 1;
    }

    int keep_tree = contains_function(tree);
    if (keep_tree && *tree_count == *tree_capacity) {
        if (*tree_capacity == (size_t)-1 / sizeof **trees) {
            fputs("<repl>: out of memory retaining function AST\n", stderr);
            stmt_free(tree);
            return 0;
        }
        size_t capacity = *tree_capacity ? *tree_capacity * 2 : 8;
        if (capacity < *tree_capacity || capacity > (size_t)-1 / sizeof **trees) {
            fputs("<repl>: out of memory retaining function AST\n", stderr);
            stmt_free(tree);
            return 0;
        }
        Stmt **grown = hk_realloc(*trees, capacity * sizeof **trees);
        if (!grown) {
            fputs("<repl>: out of memory retaining function AST\n", stderr);
            stmt_free(tree);
            return 0;
        }
        *trees = grown;
        *tree_capacity = capacity;
    }

    interpreter->failed = 0;
    interpreter->control = 0;
    interpreter->returning = 0;
    value_free(interpreter->return_value);
    interpreter->return_value = (Value){.type = VALUE_NULL};
    interpreter_run(interpreter, tree);

    if (keep_tree) (*trees)[(*tree_count)++] = tree;
    else stmt_free(tree);
    return 1;
}

static int repl(void) {
    Interpreter interpreter;
    interpreter_init(&interpreter, "<repl>");
    Stmt **trees = NULL;
    size_t tree_count = 0, tree_capacity = 0;
    puts("HakLang 1.0\nType :help for commands.");

    char *source = NULL;
    size_t length = 0, capacity = 0;
    int running = 1;
    int status = 0;
    while (running) {
        fputs(source ? "... " : "> ", stdout);
        fflush(stdout);
        size_t line_length = 0;
        int input_oom = 0;
        char *line = read_line(stdin, &line_length, &input_oom);
        if (!line) {
            if (input_oom) {
                fputs("<repl>: out of memory reading input line\n", stderr);
                status = 1;
            } else if (source && length &&
                       !process_repl_command(&interpreter, source, length, &trees,
                                             &tree_count, &tree_capacity)) {
                status = 1;
            }
            break;
        }
        if (!source && (!strcmp(line, ":quit") || !strcmp(line, ":q"))) {
            free(line);
            break;
        }
        if (!source && !strcmp(line, ":help")) {
            puts("Enter HakLang statements; use :quit to exit.");
            free(line);
            continue;
        }
        if (!source && line_length == 0) {
            free(line);
            continue;
        }

        if (length > (size_t)-1 - 2 ||
            line_length > (size_t)-1 - length - 2) {
            fputs("<repl>: input is too large\n", stderr);
            free(line);
            status = 1;
            running = 0;
            continue;
        }
        size_t needed = length + line_length + (length ? 2 : 1);
        if (needed > capacity) {
            size_t next = capacity ? capacity : 256;
            while (next < needed) {
                if (next > (size_t)-1 / 2) {
                    next = needed;
                    break;
                }
                next *= 2;
            }
            char *grown = hk_realloc(source, next);
            if (!grown) {
                fputs("<repl>: out of memory reading command\n", stderr);
                free(line);
                status = 1;
                running = 0;
                continue;
            }
            source = grown;
            capacity = next;
        }
        if (length) source[length++] = '\n';
        memcpy(source + length, line, line_length);
        length += line_length;
        source[length] = '\0';
        free(line);

        if (needs_more(source)) continue;
        if (!process_repl_command(&interpreter, source, length, &trees,
                                  &tree_count, &tree_capacity)) {
            status = 1;
            free(source);
            source = NULL;
            length = capacity = 0;
            break;
        }
        free(source);
        source = NULL;
        length = capacity = 0;
    }

    free(source);
    interpreter_free(&interpreter);
    for (size_t i = 0; i < tree_count; ++i) stmt_free(trees[i]);
    free(trees);
    return status;
}
static char *read_file(const char*path,size_t*length){FILE*f=fopen(path,"rb");if(!f){perror(path);return NULL;}if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long z=ftell(f);rewind(f);if(z<0||(uintmax_t)z>(uintmax_t)SIZE_MAX-1){fclose(f);return NULL;}char*s=hk_malloc((size_t)z+1);if(!s){fprintf(stderr,"%s: out of memory reading source file\n",path);fclose(f);return NULL;}*length=fread(s,1,(size_t)z,f);if(ferror(f)){free(s);fclose(f);return NULL;}fclose(f);s[*length]=0;return s;}
int main(int argc, char **argv) {
#ifdef HAKLANG_TEST_ALLOC
    const char *fail_after = getenv("HAKLANG_TEST_ALLOC_AFTER");
    if (fail_after) {
        char *end = NULL;
        unsigned long long value = strtoull(fail_after, &end, 10);
        if (end != fail_after && *end == '\0' &&
            (uintmax_t)value <= (uintmax_t)SIZE_MAX)
            hk_alloc_test_fail_after((size_t)value);
    }
#endif
    if (argc == 1) return repl();
    if (argc != 2) {
        fprintf(stderr, "usage: %s [file.hk]\n", argv[0]);
        return 2;
    }
    size_t length;
    char *source = read_file(argv[1], &length);
    if (!source) return 1;
    Interpreter interpreter;
    interpreter_init(&interpreter, argv[1]);
    int ok = execute(&interpreter, source, length, argv[1]);
    interpreter_free(&interpreter);
    free(source);
    return ok ? 0 : 1;
}
