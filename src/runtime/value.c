#include "value.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

static int array_reaches(const Array *from, const Array *target) {
    if (from == target) return 1;
    for (size_t i = 0; i < from->count; ++i) {
        if (from->items[i].type == VALUE_ARRAY && array_reaches(from->items[i].array, target)) return 1;
    }
    return 0;
}

Array *array_create(void) {
    Array *array = calloc(1, sizeof *array);
    if (array) array->references = 1;
    return array;
}

Value value_copy(Value value) {
    if (value.type == VALUE_STRING && value.string) {
        size_t n = strlen(value.string) + 1;
        char *copy = malloc(n);
        if (copy) memcpy(copy, value.string, n);
        value.string = copy;
    } else if (value.type == VALUE_ARRAY && value.array) {
        ++value.array->references;
    }
    return value;
}

void value_free(Value value) {
    if (value.type == VALUE_STRING) {
        free(value.string);
    } else if (value.type == VALUE_ARRAY && value.array && --value.array->references == 0) {
        for (size_t i = 0; i < value.array->count; ++i) value_free(value.array->items[i]);
        free(value.array->items);
        free(value.array);
    }
}

static int array_reserve(Array *array, size_t needed) {
    if (needed <= array->capacity) return 1;
    size_t capacity = array->capacity ? array->capacity : 4;
    while (capacity < needed) {
        if (capacity > (size_t)-1 / 2) return 0;
        capacity *= 2;
    }
    Value *items = realloc(array->items, capacity * sizeof *items);
    if (!items) return 0;
    array->items = items;
    array->capacity = capacity;
    return 1;
}

int array_push(Array *array, Value value) {
    if (value.type == VALUE_ARRAY && value.array && array_reaches(value.array, array)) return 0;
    if (!array_reserve(array, array->count + 1)) return 0;
    Value owned = value_copy(value);
    if (owned.type == VALUE_STRING && value.string && !owned.string) return 0;
    array->items[array->count++] = owned;
    return 1;
}

int array_set(Array *array, size_t index, Value value) {
    if (index >= array->count || (value.type == VALUE_ARRAY && value.array && array_reaches(value.array, array))) return 0;
    Value owned = value_copy(value);
    if (owned.type == VALUE_STRING && value.string && !owned.string) return 0;
    value_free(array->items[index]);
    array->items[index] = owned;
    return 1;
}

int array_get(const Array *array, size_t index, Value *out) {
    if (index >= array->count) return 0;
    *out = value_copy(array->items[index]);
    return !(out->type == VALUE_STRING && array->items[index].string && !out->string);
}

int array_pop(Array *array, Value *out) {
    if (!array->count) return 0;
    *out = array->items[--array->count];
    return 1;
}

char *value_string(Value value) {
    char buffer[64];
    if (value.type == VALUE_STRING) return dup(value.string ? value.string : "");
    if (value.type == VALUE_FUNCTION) return dup("<function>");
    if (value.type == VALUE_ARRAY) return dup("<array>");
    if (value.type == VALUE_NULL) return dup("null");
    if (value.type == VALUE_BOOL) return dup(value.number ? "true" : "false");
    snprintf(buffer, sizeof buffer, "%.15g", value.number);
    return dup(buffer);
}

int value_truthy(Value value) {
    return value.type == VALUE_BOOL ? value.number != 0 :
           value.type == VALUE_NUMBER ? value.number != 0 :
           value.type == VALUE_STRING ? value.string && *value.string :
           value.type == VALUE_ARRAY || value.type == VALUE_FUNCTION;
}
