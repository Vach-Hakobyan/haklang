#include "environment.h"
#include <stdlib.h>
#include <string.h>

void environment_init(Environment *env, Environment *parent) {
    env->count = 0;
    env->parent = parent;
}


Binding *environment_find_local(Environment *env, const char *name) {
    for (size_t i = 0; i < env->count; ++i) {
        if (strcmp(env->items[i].name, name) == 0) return &env->items[i];
    }
    return NULL;
}

Binding *environment_find(Environment *env, const char *name) {
    for (Environment *scope = env; scope; scope = scope->parent) {
        Binding *binding = environment_find_local(scope, name);
        if (binding) return binding;
    }
    return NULL;
}

int environment_declare(Environment *env, const char *name, Value value, int fixed) {
    if (env->count == 512 || environment_find_local(env, name)) return 0;
    size_t size = strlen(name) + 1;
    char *copy = malloc(size);
    if (!copy) return 0;
    memcpy(copy, name, size);
    Value owned = value_copy(value);
    if (owned.type == VALUE_STRING && !owned.string) {
        free(copy);
        return 0;
    }
    env->items[env->count++] = (Binding){copy, owned, fixed};
    return 1;
}

int environment_assign(Environment *env, const char *name, Value value) {
    Binding *binding = environment_find(env, name);
    if (!binding) return 0;
    if (binding->fixed) return -1;
    Value owned = value_copy(value);
    if (owned.type == VALUE_STRING && !owned.string) return 0;
    value_free(binding->value);
    binding->value = owned;
    return 1;
}

void environment_free(Environment *env) {
    for (size_t i = 0; i < env->count; ++i) {
        free(env->items[i].name);
        value_free(env->items[i].value);
    }
    env->count = 0;
    env->parent = NULL;
}
