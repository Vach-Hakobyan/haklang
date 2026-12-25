#ifndef HAKLANG_ENVIRONMENT_H
#define HAKLANG_ENVIRONMENT_H
#include "value.h"
typedef struct { char *name; Value value; int fixed; } Binding;
typedef struct Environment Environment;
struct Environment { Binding items[512]; size_t count; Environment *parent; };
void environment_init(Environment *env, Environment *parent);
int environment_declare(Environment *env,const char *name,Value value,int fixed);
Binding *environment_find_local(Environment *env,const char *name);
Binding *environment_find(Environment *env,const char *name);
/* Returns 1 on assignment, 0 when undefined, and -1 for immutable bindings. */
int environment_assign(Environment *env,const char *name,Value value);
void environment_free(Environment *env);
Value value_copy(Value v);
#endif
