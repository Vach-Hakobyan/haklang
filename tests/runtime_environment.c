#include "../src/runtime/environment.h"
#include <stdio.h>

#define CHECK(condition, message) do { if (!(condition)) { \
    fprintf(stderr, "runtime test failed: %s\n", message); return 1; \
} } while (0)

int main(void) {
    Environment global, local, nested;
    environment_init(&global, NULL);
    environment_init(&local, &global);
    environment_init(&nested, &local);
    Value ten = {VALUE_NUMBER, 10, NULL, NULL, NULL, NULL};
    Value twenty = {VALUE_NUMBER, 20, NULL, NULL, NULL, NULL};
    Value thirty = {VALUE_NUMBER, 30, NULL, NULL, NULL, NULL};

    CHECK(environment_declare(&global, "root", ten, 0) == ENVIRONMENT_DECLARED, "declare global");
    CHECK(environment_declare(&local, "local", twenty, 0) == ENVIRONMENT_DECLARED, "declare local");
    CHECK(environment_declare(&global, "shared", ten, 0) == ENVIRONMENT_DECLARED, "declare parent binding");
    CHECK(environment_declare(&local, "shared", twenty, 0) == ENVIRONMENT_DECLARED, "shadow parent binding");
    CHECK(environment_declare(&global, "locked", ten, 1) == ENVIRONMENT_DECLARED, "declare immutable binding");

    CHECK(environment_find(&global, "root")->value.number == 10, "global lookup");
    CHECK(environment_find(&local, "local")->value.number == 20, "local lookup");
    CHECK(environment_find(&nested, "root")->value.number == 10, "recursive parent lookup");
    CHECK(environment_find(&local, "shared")->value.number == 20, "local shadows parent");
    CHECK(environment_find(&global, "shared")->value.number == 10, "shadow leaves parent unchanged");
    CHECK(environment_assign(&nested, "root", thirty) == ENVIRONMENT_ASSIGNED, "assign parent binding");
    CHECK(environment_find(&global, "root")->value.number == 30, "parent assignment changed owner");
    CHECK(environment_assign(&nested, "missing", ten) == ENVIRONMENT_UNDEFINED, "undefined assignment rejected");
    CHECK(environment_find(&nested, "missing") == NULL, "undefined lookup");
    CHECK(environment_assign(&local, "locked", twenty) == ENVIRONMENT_IMMUTABLE, "immutable assignment rejected");
    CHECK(environment_find(&global, "locked")->value.number == 10, "immutable value unchanged");
    CHECK(environment_declare(&local, "root", twenty, 0) == ENVIRONMENT_DECLARED, "local declaration does not overwrite parent");
    CHECK(environment_find(&local, "root")->value.number == 20, "local shadow value visible");
    CHECK(environment_find(&global, "root")->value.number == 30, "parent retains assigned value");

    Environment limited;
    environment_init(&limited, NULL);
    for (size_t i = 0; i < HAKLANG_ENVIRONMENT_CAPACITY; ++i) {
        char name[32];
        snprintf(name, sizeof name, "binding-%zu", i);
        CHECK(environment_declare(&limited, name, ten, 0) == ENVIRONMENT_DECLARED,
              "declare through environment capacity");
    }
    CHECK(environment_declare(&limited, "one-too-many", ten, 0) == ENVIRONMENT_FULL,
          "environment capacity has an explicit limit result");
    CHECK(environment_declare(&limited, "binding-0", ten, 0) == ENVIRONMENT_DUPLICATE,
          "duplicate declaration is distinguishable at capacity");
    environment_free(&limited);

    environment_free(&nested);
    environment_free(&local);
    environment_free(&global);
    puts("Runtime environment tests passed.");
    return 0;
}
