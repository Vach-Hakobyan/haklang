#ifndef HAKLANG_ENVIRONMENT_H
#define HAKLANG_ENVIRONMENT_H
#include "value.h"
#define HAKLANG_ENVIRONMENT_CAPACITY 512
typedef struct { char *name; Value value; int fixed; } Binding;
typedef struct Environment Environment;
struct Environment { Binding items[HAKLANG_ENVIRONMENT_CAPACITY]; size_t count; Environment *parent; };
typedef enum {
    ENVIRONMENT_DECLARED,
    ENVIRONMENT_DUPLICATE,
    ENVIRONMENT_FULL,
    ENVIRONMENT_OUT_OF_MEMORY,
    ENVIRONMENT_INVALID_ARGUMENT
} EnvironmentDeclareResult;
typedef enum {
    ENVIRONMENT_ASSIGNED = 1,
    ENVIRONMENT_UNDEFINED = 0,
    ENVIRONMENT_IMMUTABLE = -1,
    ENVIRONMENT_ASSIGN_OUT_OF_MEMORY = -2,
    ENVIRONMENT_ASSIGN_INVALID_ARGUMENT = -3
} EnvironmentAssignResult;
void environment_init(Environment *env, Environment *parent);
EnvironmentDeclareResult environment_declare(Environment *env,const char *name,Value value,int fixed);
Binding *environment_find_local(Environment *env,const char *name);
Binding *environment_find(Environment *env,const char *name);
EnvironmentAssignResult environment_assign(Environment *env,const char *name,Value value);
void environment_free(Environment *env);
Value value_copy(Value v);
#endif
