#include "../utils/alloc.h"
#include "environment.h"
#include <stdlib.h>
#include <string.h>

void environment_init(Environment *env, Environment *parent) {
    if (!env) return;
    env->count = 0;
    env->parent = parent;
}


Binding *environment_find_local(Environment *env, const char *name) {
    if (!env || !name) return NULL;
    for (size_t i = 0; i < env->count; ++i) {
        if (strcmp(env->items[i].name, name) == 0) return &env->items[i];
    }
    return NULL;
}

Binding *environment_find(Environment *env, const char *name) {
    if (!name) return NULL;
    for (Environment *scope = env; scope; scope = scope->parent) {
        Binding *binding = environment_find_local(scope, name);
        if (binding) return binding;
    }
    return NULL;
}

EnvironmentDeclareResult environment_declare(Environment *env, const char *name,
                                              Value value, int fixed) {
    if (!env || !name) return ENVIRONMENT_INVALID_ARGUMENT;
    if (environment_find_local(env, name)) return ENVIRONMENT_DUPLICATE;
    if (env->count >= HAKLANG_ENVIRONMENT_CAPACITY) return ENVIRONMENT_FULL;
    size_t name_length = strlen(name);
    if (name_length == (size_t)-1) return ENVIRONMENT_OUT_OF_MEMORY;
    size_t size = name_length + 1;
    char *copy = hk_malloc(size);
    if (!copy) return ENVIRONMENT_OUT_OF_MEMORY;
    memcpy(copy, name, size);
    Value owned = value_copy(value);
    if (!value_copy_succeeded(value, owned)) {
        free(copy);
        return ENVIRONMENT_OUT_OF_MEMORY;
    }
    env->items[env->count++] = (Binding){copy, owned, fixed};
    return ENVIRONMENT_DECLARED;
}

EnvironmentAssignResult environment_assign(Environment *env, const char *name,
                                            Value value) {
    if (!env || !name) return ENVIRONMENT_ASSIGN_INVALID_ARGUMENT;
    Binding *binding = environment_find(env, name);
    if (!binding) return ENVIRONMENT_UNDEFINED;
    if (binding->fixed) return ENVIRONMENT_IMMUTABLE;
    Value owned = value_copy(value);
    if (!value_copy_succeeded(value, owned))
        return ENVIRONMENT_ASSIGN_OUT_OF_MEMORY;
    value_free(binding->value);
    binding->value = owned;
    return ENVIRONMENT_ASSIGNED;
}

void environment_free(Environment *env) {
    if (!env) return;
    for (size_t i = 0; i < env->count; ++i) {
        free(env->items[i].name);
        value_free(env->items[i].value);
    }
    env->count = 0;
    env->parent = NULL;
}
