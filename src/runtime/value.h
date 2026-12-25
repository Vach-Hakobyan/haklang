#ifndef HAKLANG_VALUE_H
#define HAKLANG_VALUE_H
#include <stddef.h>
typedef struct Array Array;
typedef enum { VALUE_NULL, VALUE_NUMBER, VALUE_BOOL, VALUE_STRING, VALUE_FUNCTION, VALUE_ARRAY } ValueType;
typedef struct { ValueType type; double number; char *string; void *function; Array *array; } Value;
struct Array { size_t references; size_t count; size_t capacity; Value *items; };
void value_free(Value value);
Value value_copy(Value value);
char *value_string(Value value);
int value_truthy(Value value);
Array *array_create(void);
int array_push(Array *array, Value value);
int array_set(Array *array, size_t index, Value value);
int array_get(const Array *array, size_t index, Value *out);
int array_pop(Array *array, Value *out);
#endif
