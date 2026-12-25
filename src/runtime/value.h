#ifndef HAKLANG_VALUE_H
#define HAKLANG_VALUE_H
#include <stddef.h>
typedef struct Array Array;
typedef struct Object Object;
typedef enum { VALUE_NULL, VALUE_NUMBER, VALUE_BOOL, VALUE_STRING, VALUE_FUNCTION, VALUE_ARRAY, VALUE_OBJECT } ValueType;
typedef struct { ValueType type; double number; char *string; void *function; Array *array; Object *object; } Value;
struct Array { size_t references; size_t count; size_t capacity; Value *items; };
typedef struct { char *key; Value value; } ObjectEntry;
struct Object { size_t references; size_t count; size_t capacity; ObjectEntry *entries; };
void value_free(Value value);
Value value_copy(Value value);
int value_copy_succeeded(Value source, Value copy);
char *value_string(Value value);
int value_truthy(Value value);
Array *array_create(void);
int array_push(Array *array, Value value);
int array_set(Array *array, size_t index, Value value);
int array_get(const Array *array, size_t index, Value *out);
int array_pop(Array *array, Value *out);
Object *object_create(void);
int object_get(const Object *object, const char *key, Value *out);
int object_set(Object *object, const char *key, Value value);
#endif
