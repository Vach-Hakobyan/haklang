#include "../src/interpreter/interpreter.h"
#include "../src/parser/parser.h"
#include "../src/runtime/environment.h"
#include "../src/utils/alloc.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { \
        fprintf(stderr, "allocation failure test failed: %s\n", message); \
        hk_alloc_test_disable(); \
        return 1; \
    } \
} while (0)

static int parser_failures(void) {
    static const char source[] =
        "make values = [1, 2, 3]\n"
        "make user = {name: \"Vach\", active: true}\n"
        "create echo(value) { give value }\n"
        "show echo(user.name)\n";
    int observed_failure = 0;
    int observed_success = 0;

    for (size_t failure = 0; failure < 128; ++failure) {
        Parser parser;
        parser_init(&parser, source, sizeof source - 1, "<alloc-test>");
        parser.suppress_diagnostics = 1;
        hk_alloc_test_fail_after(failure);
        Stmt *program = parser_program(&parser);
        size_t attempts = hk_alloc_test_attempts();
        hk_alloc_test_disable();

        if (attempts > failure) {
            CHECK(parser.failed && program == NULL,
                  "parser returned partial AST after allocation failure");
            observed_failure = 1;
        } else {
            CHECK(!parser.failed && program != NULL,
                  "parser failed after the injected allocation point");
            stmt_free(program);
            observed_success = 1;
            break;
        }
        stmt_free(program);
    }
    CHECK(observed_failure && observed_success,
          "parser allocation sweep did not cover failure and success");

    const char bounded_source[] = {'s', 'h', 'o', 'w', ' ', '1', '2'};
    Parser bounded_parser;
    parser_init(&bounded_parser, bounded_source, sizeof bounded_source,
                "<bounded-source>");
    bounded_parser.suppress_diagnostics = 1;
    Stmt *bounded_program = parser_program(&bounded_parser);
    CHECK(!bounded_parser.failed && bounded_program &&
          bounded_program->count == 1 &&
          bounded_program->items[0]->expr->number == 12,
          "number parsing stays within the supplied source length");
    stmt_free(bounded_program);
    return 0;
}

static int interpreter_failures(void) {
    static const char source[] =
        "make text = \"haklang\"\n"
        "text = text.upper() + \"!\"\n";
    Parser parser;
    parser_init(&parser, source, sizeof source - 1, "<alloc-test>");
    parser.suppress_diagnostics = 1;
    Stmt *program = parser_program(&parser);
    CHECK(!parser.failed && program, "parse interpreter allocation test");

    int observed_failure = 0;
    int observed_success = 0;
    for (size_t failure = 0; failure < 32; ++failure) {
        Interpreter interpreter;
        interpreter_init(&interpreter, "<alloc-test>");
        interpreter.suppress_diagnostics = 1;
        hk_alloc_test_fail_after(failure);
        int ok = interpreter_run(&interpreter, program);
        size_t attempts = hk_alloc_test_attempts();
        hk_alloc_test_disable();

        if (attempts > failure) {
            CHECK(!ok && interpreter.failed,
                  "interpreter ignored an injected allocation failure");
            observed_failure = 1;
        } else {
            CHECK(ok && !interpreter.failed,
                  "interpreter failed beyond its allocation count");
            observed_success = 1;
            interpreter_free(&interpreter);
            break;
        }
        interpreter_free(&interpreter);
    }
    stmt_free(program);
    CHECK(observed_failure && observed_success,
          "interpreter allocation sweep did not cover failure and success");
    return 0;
}

static int input_allocation_failure(void) {
    static const char source[] = "show ask()\n";
    Parser parser;
    parser_init(&parser, source, sizeof source - 1, "<alloc-test>");
    parser.suppress_diagnostics = 1;
    Stmt *program = parser_program(&parser);
    CHECK(!parser.failed && program, "parse input allocation test");
    Interpreter interpreter;
    interpreter_init(&interpreter, "<alloc-test>");
    interpreter.suppress_diagnostics = 1;
    hk_alloc_test_fail_after(0);
    int ok = interpreter_run(&interpreter, program);
    hk_alloc_test_disable();
    CHECK(!ok && interpreter.failed,
          "ask reports input-buffer allocation failure safely");
    interpreter_free(&interpreter);
    stmt_free(program);
    return 0;
}

static int runtime_failures(void) {
    hk_alloc_test_fail_after(0);
    CHECK(array_create() == NULL, "array creation reports allocation failure");
    hk_alloc_test_disable();

    hk_alloc_test_fail_after(0);
    CHECK(object_create() == NULL, "object creation reports allocation failure");
    hk_alloc_test_disable();

    Array *saturated_array = array_create();
    Array *array_owner = array_create();
    if (!saturated_array || !array_owner) {
        value_free((Value){.type = VALUE_ARRAY, .array = saturated_array});
        value_free((Value){.type = VALUE_ARRAY, .array = array_owner});
        CHECK(0, "create arrays for retain overflow test");
    }
    saturated_array->references = SIZE_MAX;
    CHECK(!array_push(array_owner,
                      (Value){.type = VALUE_ARRAY, .array = saturated_array}) &&
          array_owner->count == 0,
          "array retain rejects reference-count overflow");
    saturated_array->references = 1;
    value_free((Value){.type = VALUE_ARRAY, .array = saturated_array});
    value_free((Value){.type = VALUE_ARRAY, .array = array_owner});

    Object *saturated_object = object_create();
    Object *object_owner = object_create();
    if (!saturated_object || !object_owner) {
        value_free((Value){.type = VALUE_OBJECT, .object = saturated_object});
        value_free((Value){.type = VALUE_OBJECT, .object = object_owner});
        CHECK(0, "create objects for retain overflow test");
    }
    saturated_object->references = SIZE_MAX;
    CHECK(!object_set(object_owner, "nested",
                      (Value){.type = VALUE_OBJECT, .object = saturated_object}) &&
          object_owner->count == 0,
          "object retain rejects reference-count overflow");
    saturated_object->references = 1;
    value_free((Value){.type = VALUE_OBJECT, .object = saturated_object});
    value_free((Value){.type = VALUE_OBJECT, .object = object_owner});

    Array *array = array_create();
    CHECK(array != NULL, "create array for push failure tests");
    Value string = {.type = VALUE_STRING, .string = "value"};
    hk_alloc_test_fail_after(0);
    CHECK(!array_push(array, string) && array->count == 0,
          "array push preserves state when growth fails");
    hk_alloc_test_disable();
    CHECK(array_push(array, string), "populate array before copy failure test");
    hk_alloc_test_fail_after(0);
    CHECK(!array_set(array, 0, string) && array->count == 1,
          "array set preserves old value when string copy fails");
    hk_alloc_test_disable();
    Value retrieved;
    hk_alloc_test_fail_after(0);
    CHECK(!array_get(array, 0, &retrieved) && retrieved.type == VALUE_STRING &&
          retrieved.string == NULL,
          "array get reports retained string allocation failure");
    hk_alloc_test_disable();
    value_free((Value){.type = VALUE_ARRAY, .array = array});

    Object *object = object_create();
    CHECK(object != NULL, "create object for set failure tests");
    hk_alloc_test_fail_after(0);
    CHECK(!object_set(object, "key", string) && object->count == 0,
          "object set handles value-copy failure");
    hk_alloc_test_disable();
    hk_alloc_test_fail_after(1);
    CHECK(!object_set(object, "key", string) && object->count == 0,
          "object set handles key allocation failure");
    hk_alloc_test_disable();
    hk_alloc_test_fail_after(1);
    CHECK(!object_set(object, "key", (Value){.type = VALUE_NUMBER, .number = 1}) &&
          object->count == 0, "object set handles entry growth failure");
    hk_alloc_test_disable();
    CHECK(object_set(object, "key", string), "store string before object get failure");
    hk_alloc_test_fail_after(0);
    CHECK(!object_get(object, "key", &retrieved) && retrieved.type == VALUE_STRING &&
          retrieved.string == NULL,
          "object get reports retained string allocation failure");
    hk_alloc_test_disable();
    value_free((Value){.type = VALUE_OBJECT, .object = object});

    char *formatted;
    hk_alloc_test_fail_after(0);
    formatted = value_string(string);
    CHECK(formatted == NULL, "value_string reports allocation failure");
    hk_alloc_test_disable();

    Environment environment;
    environment_init(&environment, NULL);
    Object *saturated_binding = object_create();
    CHECK(saturated_binding != NULL, "create object for environment retain test");
    saturated_binding->references = SIZE_MAX;
    CHECK(environment_declare(&environment, "object",
                              (Value){.type = VALUE_OBJECT,
                                      .object = saturated_binding}, 0) ==
              ENVIRONMENT_OUT_OF_MEMORY && environment.count == 0,
          "environment declaration reports failed container retain");
    saturated_binding->references = 1;
    value_free((Value){.type = VALUE_OBJECT, .object = saturated_binding});
    hk_alloc_test_fail_after(0);
    CHECK(environment_declare(&environment, "name", string, 0) == ENVIRONMENT_OUT_OF_MEMORY,
          "environment declaration handles name allocation failure");
    hk_alloc_test_disable();
    hk_alloc_test_fail_after(1);
    CHECK(environment_declare(&environment, "name", string, 0) == ENVIRONMENT_OUT_OF_MEMORY &&
          environment.count == 0,
          "environment declaration handles binding value copy failure");
    hk_alloc_test_disable();
    CHECK(environment_declare(&environment, "name", string, 0) == ENVIRONMENT_DECLARED,
          "declare string before binding copy failure");
    hk_alloc_test_fail_after(0);
    CHECK(environment_assign(&environment, "name", string) ==
          ENVIRONMENT_ASSIGN_OUT_OF_MEMORY,
          "environment assignment reports string copy failure");
    hk_alloc_test_disable();
    CHECK(strcmp(environment_find(&environment, "name")->value.string, "value") == 0,
          "failed environment assignment preserves the old value");
    environment_free(&environment);
    return 0;
}

int main(void) {
    CHECK(runtime_failures() == 0, "Runtime allocation checks");
    CHECK(parser_failures() == 0, "Parser and AST allocation checks");
    CHECK(interpreter_failures() == 0, "Interpreter string allocation checks");
    CHECK(input_allocation_failure() == 0, "input allocation checks");
    puts("Allocation failure tests passed.");
    return 0;
}
